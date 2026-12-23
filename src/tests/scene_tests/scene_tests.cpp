#include "tests/scene_tests/scene_tests.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

tests::scene_test_types tests::scene_test_register ( world::world& into ) {

	scene_test_types made;
	world::type_record label;
	world::type_record aim;
	stock::text why;

	world::world_start ( into );
	made.base = world_test_register ( into );
	label.name = stock::text ( "label" );
	label.size = 16;
	label.align = 8;
	label.fields.push ( world::field_make ( "name", world::field_kind::TEXT, 0 ) );
	label.fields.push ( world::field_make ( "blob", world::field_kind::BUFFER, 8 ) );
	aim.name = stock::text ( "aim" );
	aim.size = 16;
	aim.align = 8;
	aim.fields.push ( world::field_make ( "target", world::field_kind::ENTITY, 0 ) );
	aim.fields.push ( world::field_make ( "steps", world::field_kind::INT16, 8, 3 ) );
	world::types_add ( into.types, label, made.label, why );
	world::types_add ( into.types, aim, made.aim, why );

	return made;

}

void tests::scene_test_fill ( world::world& game, const scene_test_types& types ) {

	world::entity a = world::world_create_with ( game, &types.base.health, 1 );
	world::entity b = world::world_create_with ( game, &types.base.spot, 1 );
	world::entity c = world::world_create ( game );
	uint8_t* health = world::world_write ( game, a, types.base.health );
	float amount = 1.5f;
	uint16_t armor = 3;
	const float where [ 3 ] = { 1.0f, -2.25f, 0.1f };
	int32_t floor = -4;

	health [ 0 ] = 1;
	stock::bytes_copy ( health + 4, &amount, 4 );
	stock::bytes_copy ( health + 8, &armor, 2 );
	stock::bytes_copy ( world::world_write ( game, b, types.base.spot ), where, 12 );
	stock::bytes_copy ( world::world_write ( game, b, types.base.spot ) + 12, &floor, 4 );
	world::world_add ( game, b, types.base.player );
	world::world_add ( game, c, types.base.turn );

	uint8_t* label = world::world_add ( game, c, types.label );
	world::store_handle name;
	world::store_handle blob = world::store_make ( game.data, 3 );
	const uint8_t bytes [ 3 ] = { 0xDE, 0xAD, 0x01 };

	world::store_text_set ( game.data, name, "the \"third\" one" );
	stock::bytes_copy ( world::store_bytes ( game.data, blob ), bytes, 3 );
	stock::bytes_copy ( label, &name, 8 );
	stock::bytes_copy ( label + 8, &blob, 8 );

	uint8_t* aim = world::world_add ( game, a, types.aim );
	const int16_t steps [ 3 ] = { 1, -2, 3 };

	stock::bytes_copy ( aim, &c, 8 );
	stock::bytes_copy ( aim + 8, steps, 6 );
	world::hierarchy_set_parent ( game, b, a, 2 );
	world::hierarchy_set_parent ( game, c, a, 1 );

}

stock::text tests::scene_text ( const world::world& game ) {

	stock::lines_writer out;

	world::scene_write ( game, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

int32_t tests::scene_lines_differing ( const char* a, const char* b ) {

	int32_t differing = 0;
	int32_t i = 0;
	int32_t j = 0;
	int32_t size_a = stock::length ( a );
	int32_t size_b = stock::length ( b );

	while ( i < size_a || j < size_b ) {

		int32_t end_a = i;
		int32_t end_b = j;

		while ( end_a < size_a && a [ end_a ] != '\n' )
			end_a++;

		while ( end_b < size_b && b [ end_b ] != '\n' )
			end_b++;

		bool same = end_a - i == end_b - j && stock::bytes_equal ( a + i, b + j, end_a - i );

		differing += same ? 0 : 1;
		i = end_a + 1;
		j = end_b + 1;

	}

	return differing;

}

void tests::scene_lines_round_trip_a_world ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );

	scene_test_fill ( game, types );

	stock::text written = scene_text ( game );

	report.expect ( written.starts ( "lathe scene 1\n@0 entity\n" ), "a scene starts with its header and the first entity" );
	report.expect ( written.find ( "@0 health.amount 1.5\n" ) >= 0 && written.find ( "@1 spot.where 1.0 -2.25 0.1\n" ) >= 0 && written.find ( "@1 player\n" ) >= 0, "one fact per line, records flattened, tags by name" );
	report.expect ( written.find ( "@0 aim.target @2\n" ) >= 0 && written.find ( "@0 aim.steps 1 -2 3\n" ) >= 0 && written.find ( "@1 parent.entity @0\n" ) >= 0, "links as references, arrays as runs of values" );
	report.expect ( written.find ( "@2 label.name \"the \\\"third\\\" one\"\n" ) >= 0 && written.find ( "@2 label.blob \"dead01\"\n" ) >= 0, "texts quoted and buffers in hex" );
	report.expect ( written.find ( "children" ) < 0 && written.find ( "world_transform" ) < 0, "derived lists and frame state are not saved" );

	world::world fresh;
	scene_test_types fresh_types = scene_test_register ( fresh );
	stock::text why;

	if ( !report.expect ( world::scene_read ( fresh, written.get ( ), written.size ( ), why ), why.get ( ) ) )
		return;

	report.same ( scene_text ( fresh ), written.get ( ), "reading and writing again gives the same text" );

	const world::entity* children = nullptr;
	world::entity root = world::entities_at ( fresh.entities, 0 );

	report.expect ( world::hierarchy_children ( fresh, root, children ) == 2 && children [ 0 ].index == 2 && children [ 1 ].index == 1 && fresh_types.aim != TYPES_NONE, "children lists are rebuilt from the parent links in sibling order" );

}

void tests::scene_lines_change_one_line_per_fact ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );

	scene_test_fill ( game, types );

	stock::text before = scene_text ( game );
	world::entity first = world::entities_at ( game.entities, 0 );
	float amount = 2.0f;

	stock::bytes_copy ( world::world_write ( game, first, types.base.health ) + 4, &amount, 4 );
	report.same ( scene_lines_differing ( before.get ( ), scene_text ( game ).get ( ) ), 1, "changing one field changes one line" );

}

void tests::scene_lines_refuse_bad_scenes ( check& report ) {

	auto refused = [ ] ( const char* letters, const char* wanted ) {

		world::world game;
		stock::text why;

		scene_test_register ( game );

		return !world::scene_read ( game, letters, stock::length ( letters ), why ) && why.find ( wanted ) >= 0;

	};

	report.expect ( refused ( "@0 entity\n", "lathe scene 1" ), "a scene without its header" );
	report.expect ( refused ( "lathe scene 1\n@0 nothing.at_all 1\n", "line 2" ), "an unknown type, with its line" );
	report.expect ( refused ( "lathe scene 1\n@0 health.missing 1\n", "field" ), "an unknown field" );
	report.expect ( refused ( "lathe scene 1\n@0 health.amount \"x\"\n", "number" ), "a value of the wrong kind" );
	report.expect ( refused ( "lathe scene 1\n@0 health.armor 70000\n", "fit" ), "a whole number too large for its field" );
	report.expect ( refused ( "lathe scene 1\n@0 health.alive yes\n", "true or false" ), "a truth that is not true or false" );
	report.expect ( refused ( "lathe scene 1\n@0 health.amount 1 2\n", "more values" ), "more values than the field holds" );
	report.expect ( refused ( "lathe scene 1\n@0 spot.where 1 2\n", "missing" ), "fewer values than the field holds" );
	report.expect ( refused ( "lathe scene 1\n@0 aim.target @9\n", "not in the scene" ), "a link to an entity the scene does not have" );
	report.expect ( refused ( "lathe scene 1\n@0 children.list \"00\"\n", "not registered for scenes" ), "a derived component" );
	report.expect ( refused ( "lathe scene 1\nentity\n", "line 2" ), "a line not starting with an entity" );
	report.expect ( refused ( "lathe scene 1\n@1 entity\n@1 parent.entity @1\n@1 parent.order 0\n", "loop" ), "an entity that is its own parent" );
	report.expect ( refused ( "lathe scene 1\n@1 entity\n@1 parent.entity @3\n@1 parent.order 0\n@2 entity\n@2 parent.entity @1\n@2 parent.order 0\n@3 entity\n@3 parent.entity @2\n@3 parent.order 0\n", "loop" ), "parents that come back around, which would hide them all from the hierarchy" );

}

void tests::scene_lines_hold_whole_numbers_to_their_fields ( check& report ) {

	const scene_test_limits all [ ] = {
		{ world::field_kind::INT8, { "-128", "127", "-129", "128" } },
		{ world::field_kind::UINT8, { "0", "255", "-1", "256" } },
		{ world::field_kind::INT16, { "-32768", "32767", "-32769", "32768" } },
		{ world::field_kind::UINT16, { "0", "65535", "-1", "65536" } },
		{ world::field_kind::INT32, { "-2147483648", "2147483647", "-2147483649", "2147483648" } },
		{ world::field_kind::UINT32, { "0", "4294967295", "-1", "4294967296" } },
		{ world::field_kind::ENUM, { "-2147483648", "2147483647", "-2147483649", "2147483648" } }
	};

	for ( const scene_test_limits& one : all ) {

		for ( int32_t i = 0; i < 4; i++ ) {

			world::world game;
			world::type_record whole;
			stock::text why;
			int32_t type = TYPES_NONE;
			bool inside = i < 2;

			world::world_start ( game );
			whole.name = stock::text ( "whole" );
			whole.size = 8;
			whole.align = 8;
			whole.fields.push ( world::field_make ( "value", one.kind, 0 ) );
			world::types_add ( game.types, whole, type, why );

			stock::text scene = stock::writer ( ).add ( "lathe scene 1\n@0 entity\n@0 whole.value " ).add ( one.numbers [ i ] ).add ( "\n" ).take ( );
			bool fine = world::scene_read ( game, scene.get ( ), scene.size ( ), why );

			report.expect ( fine == inside && ( inside ? scene_text ( game ) == scene : why.find ( "does not fit" ) >= 0 ), scene.get ( ) );

		}

	}

}

void tests::scene_tests ( suite& into ) {

	into.add ( "scene_lines_round_trip_a_world", scene_lines_round_trip_a_world );
	into.add ( "scene_lines_change_one_line_per_fact", scene_lines_change_one_line_per_fact );
	into.add ( "scene_lines_refuse_bad_scenes", scene_lines_refuse_bad_scenes );
	into.add ( "scene_lines_hold_whole_numbers_to_their_fields", scene_lines_hold_whole_numbers_to_their_fields );

}