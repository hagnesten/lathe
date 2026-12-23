#include "tests/patterns_tests/patterns_tests.h"
#include "world/commands/commands.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"

const char* tests::patterns_crate ( int32_t version ) {

	if ( version == 2 )
		return
			"lathe scene 1\n"
			"@10 entity\n@10 health.alive true\n@10 health.amount 6\n@10 health.armor 2\n"
			"@11 entity\n@11 aim.target @10\n@11 aim.steps 1 2 3\n@11 label.name \"lid\"\n@11 parent.entity @10\n@11 parent.order 0\n@11 spot.floor 3\n"
			"@12 entity\n@12 health.amount 1\n@12 parent.entity @10\n@12 parent.order 1\n";

	if ( version == 3 )
		return
			"lathe scene 1\n"
			"@10 entity\n@10 health.alive true\n@10 health.amount 6\n@10 health.armor 2\n"
			"@11 entity\n@11 aim.target @10\n@11 aim.steps 1 2 3\n@11 label.name \"lid\"\n@11 parent.entity @10\n@11 parent.order 0\n@11 spot.floor 3\n";

	return
		"lathe scene 1\n"
		"@10 entity\n@10 health.alive true\n@10 health.amount 5\n@10 health.armor 1\n"
		"@11 entity\n@11 aim.target @10\n@11 aim.steps 1 2 3\n@11 label.name \"lid\"\n@11 parent.entity @10\n@11 parent.order 0\n@11 spot.floor 0\n";

}

float tests::patterns_amount ( const world::world& game, const scene_test_types& types, world::entity one ) {

	const uint8_t* cell = world::world_has ( game, one, types.base.health ) ? world::world_read ( game, one, types.base.health ) : nullptr;
	float amount = -1.0f;

	if ( cell )
		stock::bytes_copy ( &amount, cell + 4, 4 );

	return amount;

}

int32_t tests::patterns_armor ( const world::world& game, const scene_test_types& types, world::entity one ) {

	const uint8_t* cell = world::world_has ( game, one, types.base.health ) ? world::world_read ( game, one, types.base.health ) : nullptr;
	uint16_t armor = 0;

	if ( cell )
		stock::bytes_copy ( &armor, cell + 8, 2 );

	return cell ? armor : -1;

}

world::entity tests::patterns_child ( const world::world& game, world::entity parent ) {

	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( game, parent, children );

	return count > 0 && children ? children [ 0 ] : world::entity ( );

}

stock::text tests::patterns_label ( const world::world& game, const scene_test_types& types, world::entity one ) {

	const uint8_t* cell = world::world_has ( game, one, types.label ) ? world::world_read ( game, one, types.label ) : nullptr;
	world::store_handle name;

	if ( !cell )
		return stock::text ( );

	stock::bytes_copy ( &name, cell, 8 );

	return stock::text ( world::store_text ( game.data, name ) );

}

void tests::patterns_set_amount ( world::world& game, const scene_test_types& types, world::entity one, float amount ) {

	uint8_t* cell = world::world_write ( game, one, types.base.health );

	if ( cell )
		stock::bytes_copy ( cell + 4, &amount, 4 );

}

void tests::patterns_place_trees ( check& report ) {

	world::world game;
	world::scene_set set;
	world::pattern_library library;
	scene_test_types types = scene_test_register ( game );
	stock::text why;
	const char* crate = patterns_crate ( 1 );

	world::scenes_start ( set, 21 );
	world::patterns_start ( library, game, 5 );

	uint32_t scene = world::scenes_open ( set, "level" );

	report.expect ( world::patterns_add ( library, "crate", crate, stock::length ( crate ), why ), why.empty ( ) ? "a pattern is added from its scene text" : why.get ( ) );

	world::entity a = world::patterns_place ( game, set, scene, library, "crate", why );
	world::entity b = world::patterns_place ( game, set, scene, library, "crate", why );

	report.expect ( a.valid ( ) && b.valid ( ) && !( a == b ) && world::world_count ( game ) == 4 && world::scenes_count ( game, scene ) == 4, "placing it twice makes two trees of two entities in the scene" );

	world::entity under_a = patterns_child ( game, a );
	world::entity under_b = patterns_child ( game, b );
	world::entity target;

	if ( under_a.valid ( ) )
		stock::bytes_copy ( &target, world::world_read ( game, under_a, types.aim ), 8 );

	report.expect ( under_a.valid ( ) && under_b.valid ( ) && target == a, "each child sits under its own root and its link points inside its own tree" );
	report.expect ( patterns_label ( game, types, under_b ) == "lid" && patterns_amount ( game, types, a ) == 5.0f, "text and numbers are copied" );

	world::pattern_tag tag;

	report.expect ( world::patterns_tag ( game, under_a, tag ) && tag.pattern == stock::hash_of ( stock::text ( "crate" ) ) && tag.source == 11 && tag.instance == world::scene_key ( game, a ) && tag.overrides.empty ( ), "each member remembers its pattern, its source and its instance" );
	report.expect ( world::scene_key ( game, a ) != 10 && world::scene_key ( game, a ) != world::scene_key ( game, b ), "placed entities get fresh ids" );
	report.expect ( !world::patterns_place ( game, set, scene, library, "barrel", why ).valid ( ) && !why.empty ( ), "an unknown pattern is refused" );

}

void tests::patterns_keep_overrides_through_changes ( check& report ) {

	world::world game;
	world::scene_set set;
	world::pattern_library library;
	scene_test_types types = scene_test_register ( game );
	stock::text why;
	const char* crate = patterns_crate ( 1 );
	const char* second = patterns_crate ( 2 );
	const char* third = patterns_crate ( 3 );

	world::scenes_start ( set, 22 );
	world::patterns_start ( library, game, 6 );

	uint32_t scene = world::scenes_open ( set, "level" );

	world::patterns_add ( library, "crate", crate, stock::length ( crate ), why );

	world::entity a = world::patterns_place ( game, set, scene, library, "crate", why );
	world::entity b = world::patterns_place ( game, set, scene, library, "crate", why );

	patterns_set_amount ( game, types, a, 9.0f );
	report.expect ( world::patterns_update ( game, set, library, "crate", second, stock::length ( second ), why ), why.empty ( ) ? "the pattern changes" : why.get ( ) );
	report.expect ( patterns_amount ( game, types, a ) == 9.0f && patterns_armor ( game, types, a ) == 2, "an instance keeps the field it changed and takes the others" );
	report.expect ( patterns_amount ( game, types, b ) == 6.0f && patterns_armor ( game, types, b ) == 2, "an instance that changed nothing takes every change" );

	world::pattern_tag tag;

	world::patterns_tag ( game, a, tag );
	report.expect ( world::patterns_overridden ( tag, "health.amount" ) && !world::patterns_overridden ( tag, "health.armor" ), "the changed field is noted as an override" );

	const world::entity* children = nullptr;

	report.expect ( world::world_count ( game ) == 6 && world::hierarchy_children ( game, a, children ) == 2 && world::hierarchy_children ( game, b, children ) == 2, "an entity added to the pattern appears in every instance, under its root" );

	world::entity child = patterns_child ( game, b );
	const uint8_t* spot = child.valid ( ) && world::world_has ( game, child, types.base.spot ) ? world::world_read ( game, child, types.base.spot ) : nullptr;
	int32_t floor = -1;

	if ( spot )
		stock::bytes_copy ( &floor, spot + 12, 4 );

	report.same ( floor, 3, "changes reach the children too" );
	report.expect ( world::patterns_update ( game, set, library, "crate", third, stock::length ( third ), why ) && world::world_count ( game ) == 4, "an entity taken out of the pattern leaves every instance" );
	const char* broken = "lathe scene 1\n@10 nonsense 1\n";

	report.expect ( !world::patterns_update ( game, set, library, "crate", broken, stock::length ( broken ), why ) && world::world_count ( game ) == 4, "a broken change is refused and the pattern stays as it was" );

	stock::lines_writer kept;

	world::patterns_save ( library, "crate", kept );
	report.expect ( stock::text ( kept.out.get ( ) ).find ( "@10 health.amount 6" ) >= 0, "the library still holds the last good pattern" );

}

void tests::patterns_revert_and_apply ( check& report ) {

	world::world game;
	world::scene_set set;
	world::pattern_library library;
	scene_test_types types = scene_test_register ( game );
	stock::text why;
	const char* crate = patterns_crate ( 1 );

	world::scenes_start ( set, 23 );
	world::patterns_start ( library, game, 7 );

	uint32_t scene = world::scenes_open ( set, "level" );

	world::patterns_add ( library, "crate", crate, stock::length ( crate ), why );

	world::entity a = world::patterns_place ( game, set, scene, library, "crate", why );
	world::entity b = world::patterns_place ( game, set, scene, library, "crate", why );

	patterns_set_amount ( game, types, a, 9.0f );
	report.same ( world::patterns_detect ( game, library, stock::hash_of ( stock::text ( "crate" ) ) ), 1, "a changed field is found by comparing with the pattern" );
	report.expect ( world::patterns_revert ( game, library, a, "health.amount" ) && patterns_amount ( game, types, a ) == 5.0f, "reverting puts the pattern's value back" );

	world::pattern_tag tag;

	world::patterns_tag ( game, a, tag );
	report.expect ( tag.overrides.empty ( ) && !world::patterns_revert ( game, library, a, "health.amount" ), "and forgets the override" );

	world::entity lid = patterns_child ( game, b );
	uint8_t* label = world::world_write ( game, lid, types.label );
	world::store_handle name;
	uint16_t armor = 7;

	stock::bytes_copy ( &name, label, 8 );
	world::store_text_set ( game.data, name, "box" );
	stock::bytes_copy ( world::world_write ( game, lid, types.label ), &name, 8 );
	stock::bytes_copy ( world::world_write ( game, b, types.base.health ) + 8, &armor, 2 );
	patterns_set_amount ( game, types, a, 9.0f );

	report.expect ( world::patterns_apply ( game, set, library, lid, why ), why.empty ( ) ? "an instance's changes are applied to the pattern" : why.get ( ) );
	report.expect ( patterns_armor ( game, types, a ) == 7 && patterns_label ( game, types, patterns_child ( game, a ) ) == "box", "the other instance takes them" );
	report.expect ( patterns_amount ( game, types, a ) == 9.0f, "but keeps its own override" );

	stock::lines_writer written;

	world::patterns_save ( library, "crate", written );

	stock::text saved ( written.out.get ( ), written.out.size ( ) );

	report.expect ( saved.find ( "@10 health.armor 7" ) >= 0 && saved.find ( "@11 label.name \"box\"" ) >= 0 && saved.find ( "health.amount 9" ) < 0, "the pattern saves with the applied values and without the other instance's override" );

	world::patterns_tag ( game, b, tag );
	report.expect ( tag.overrides.empty ( ), "the applied instance has no overrides left" );

}

void tests::patterns_nest_and_vary ( check& report ) {

	world::world game;
	world::scene_set set;
	world::pattern_library library;
	scene_test_types types = scene_test_register ( game );
	stock::text why;
	const char* wheel = "lathe scene 1\n@20 entity\n@20 health.amount 1\n";
	const char* wheel_two = "lathe scene 1\n@20 entity\n@20 health.amount 2\n";
	const char* cart = "lathe scene 1\n@30 entity\n@30 spot.floor 0\n";

	world::scenes_start ( set, 24 );
	world::patterns_start ( library, game, 8 );

	uint32_t scene = world::scenes_open ( set, "level" );

	world::patterns_add ( library, "wheel", wheel, stock::length ( wheel ), why );
	world::patterns_add ( library, "cart", cart, stock::length ( cart ), why );
	report.expect ( world::patterns_nest ( library, "cart", "wheel", why ).valid ( ), "a wheel is placed inside the cart pattern" );
	report.expect ( world::patterns_variant ( library, "cart", "red_cart", why ), "a red cart is made as a variant of the cart" );

	const world::pattern_entry* red = world::patterns_entry ( library, "red_cart" );
	world::entity red_root = red ? world::patterns_root ( library, *red ) : world::entity ( );
	int32_t five = 5;

	if ( red_root.valid ( ) )
		stock::bytes_copy ( world::world_write ( *library.store, red_root, types.base.spot ) + 12, &five, 4 );

	world::entity placed = world::patterns_place ( game, set, scene, library, "red_cart", why );
	world::entity inner = patterns_child ( game, placed );
	int32_t floor = -1;

	if ( placed.valid ( ) )
		stock::bytes_copy ( &floor, world::world_read ( game, placed, types.base.spot ) + 12, 4 );

	report.expect ( floor == 5 && inner.valid ( ) && patterns_amount ( game, types, inner ) == 1.0f, "the variant places with its own value and the nested wheel" );
	report.expect ( world::patterns_update ( game, set, library, "wheel", wheel_two, stock::length ( wheel_two ), why ), "the wheel changes" );

	inner = patterns_child ( game, placed );
	stock::bytes_copy ( &floor, world::world_read ( game, placed, types.base.spot ) + 12, 4 );
	report.expect ( patterns_amount ( game, types, inner ) == 2.0f, "the change runs from the wheel through the cart and the variant into the placed instance" );
	report.same ( floor, 5, "while the variant keeps its own value" );

	stock::lines_writer saved_cart;
	world::pattern_library again;
	world::world other;

	world::patterns_save ( library, "cart", saved_cart );
	scene_test_register ( other );
	world::patterns_start ( again, other, 9 );
	world::patterns_add ( again, "wheel", wheel_two, stock::length ( wheel_two ), why );
	report.expect ( world::patterns_add ( again, "cart", saved_cart.out.get ( ), saved_cart.out.size ( ), why ), why.empty ( ) ? "a saved nested pattern reads back" : why.get ( ) );

	stock::list < uint64_t > chain;

	world::patterns_dependents ( again, stock::hash_of ( stock::text ( "wheel" ) ), chain );
	report.expect ( chain.count ( ) == 1 && chain [ 0 ] == stock::hash_of ( stock::text ( "cart" ) ), "and still knows it holds a wheel" );

}

void tests::patterns_spawn_while_the_world_runs ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		world::world authored;
		world::world game;

		scene_test_register ( authored );

		scene_test_types types = scene_test_register ( game );

		world::patterns_offer ( authored, stock::text ( "crate" ), stock::text ( patterns_crate ( 1 ) ) );
		world::patterns_offer ( authored, stock::text ( "torn" ), stock::text ( "lathe scene 1\n@10 health.amount\n" ) );
		world::patterns_offer ( authored, stock::text ( "crate" ), stock::text ( patterns_crate ( 2 ) ) );
		world::patterns_share ( authored, game );

		const world::pattern_entry* crate = world::patterns_ready ( game, "crate" );

		if ( !report.expect ( crate && crate->parts.count ( ) == 3 && !world::patterns_ready ( game, "torn" ) && !world::patterns_ready ( game, "barrel" ), "a running world gets the newest text of each pattern, and only those that read" ) )
			return;

		report.expect ( game.pattern_files.count ( ) == 2 && !game.pattern_files [ 1 ].problem.empty ( ), "one that does not read keeps the reason" );

		world::command_list first;
		world::command_list second;
		uint8_t health [ 12 ] = { };
		float nine = 9.0f;

		stock::bytes_copy ( health + 4, &nine, 4 );
		world::commands_at ( first, 1, 0, 0 );
		world::commands_place ( first, crate->key );
		world::commands_at ( second, 2, 0, 0 );

		world::entity fresh = world::commands_place ( second, crate->key );

		world::commands_set ( second, fresh, types.base.health, health, 12 );
		world::commands_place ( second, 77 );
		world::commands_join ( first, second );

		world::command_list* lists [ 1 ] = { &first };

		world::commands_apply ( game, lists, 1 );

		int32_t roots = 0;
		int32_t changed = 0;
		bool whole = true;

		for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

			world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );
			const world::entity* children = nullptr;

			if ( !one.valid ( ) || world::hierarchy_parent ( game, one ).valid ( ) )
				continue;

			world::entity lid = patterns_child ( game, one );
			world::entity target;

			if ( lid.valid ( ) )
				stock::bytes_copy ( &target, world::world_read ( game, lid, types.aim ), 8 );

			roots++;
			changed += patterns_amount ( game, types, one ) == 9.0f;
			whole = whole && world::hierarchy_children ( game, one, children ) == 2 && target == one && patterns_label ( game, types, lid ) == "lid";

		}

		report.expect ( world::world_count ( game ) == 6 && roots == 2 && whole, "each copy has all its parts, linked among themselves" );
		report.expect ( changed == 1, "a command after it in the same tick changes only its own copy" );
		hashes [ round ] = world::snapshot_hash ( game );

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ] && hashes [ 0 ] != 0, "and the same commands make the same world" );

}

void tests::patterns_tests ( suite& into ) {

	into.add ( "patterns_place_trees", patterns_place_trees );
	into.add ( "patterns_keep_overrides_through_changes", patterns_keep_overrides_through_changes );
	into.add ( "patterns_revert_and_apply", patterns_revert_and_apply );
	into.add ( "patterns_nest_and_vary", patterns_nest_and_vary );
	into.add ( "patterns_spawn_while_the_world_runs", patterns_spawn_while_the_world_runs );

}