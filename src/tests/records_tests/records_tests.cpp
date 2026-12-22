#include "tests/records_tests/records_tests.h"
#include "stock/memory/bytes/bytes.h"

stock::text tests::records_json ( const world::world& game, int32_t type, const uint8_t* cell ) {

	stock::json_writer out;

	world::record_write ( game, *world::types_at ( game.types, type ), cell, out );

	return out.out.take ( );

}

bool tests::records_take ( world::world& game, int32_t type, uint8_t* cell, const char* letters, stock::text& why, bool extras ) {

	stock::json_document document;

	if ( !stock::json_read ( letters, stock::length ( letters ), document ) ) {

		why = document.problem;

		return false;

	}

	return world::record_read ( game, *world::types_at ( game.types, type ), cell, document, 0, why, extras );

}

void tests::records_write_components_as_json ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );

	scene_test_fill ( game, types );

	world::entity a = world::entities_at ( game.entities, 0 );
	world::entity b = world::entities_at ( game.entities, 1 );
	world::entity c = world::entities_at ( game.entities, 2 );

	report.same ( records_json ( game, types.base.health, world::world_read ( game, a, types.base.health ) ), "{\"alive\":true,\"amount\":1.5,\"armor\":3}", "truths and numbers by field name" );
	report.same ( records_json ( game, types.base.spot, world::world_read ( game, b, types.base.spot ) ), "{\"where\":{\"x\":1.0,\"y\":-2.25,\"z\":0.1},\"floor\":-4}", "a vector as an object, floats in their fewest digits" );
	report.same ( records_json ( game, types.aim, world::world_read ( game, a, types.aim ) ), "{\"target\":2,\"steps\":[1,-2,3]}", "a link as the entity's id, several values as a list" );
	report.same ( records_json ( game, types.label, world::world_read ( game, c, types.label ) ), "{\"name\":\"the \\\"third\\\" one\",\"blob\":\"dead01\"}", "text escaped and a buffer in hex" );

}

void tests::records_come_back_the_same ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );
	stock::text why;

	scene_test_fill ( game, types );

	world::entity a = world::entities_at ( game.entities, 0 );
	world::entity c = world::entities_at ( game.entities, 2 );
	stock::text before = scene_text ( game );
	stock::text aim = records_json ( game, types.aim, world::world_read ( game, a, types.aim ) );
	stock::text label = records_json ( game, types.label, world::world_read ( game, c, types.label ) );

	report.expect ( records_take ( game, types.aim, world::world_write ( game, a, types.aim ), "{\"target\":null,\"steps\":[0,0,0]}", why ), why.get ( ) );
	report.expect ( records_take ( game, types.label, world::world_write ( game, c, types.label ), "{\"name\":\"\",\"blob\":\"\"}", why ), why.get ( ) );
	report.expect ( scene_text ( game ) != before, "the components are changed" );
	report.expect ( records_take ( game, types.aim, world::world_write ( game, a, types.aim ), aim.get ( ), why ), why.get ( ) );
	report.expect ( records_take ( game, types.label, world::world_write ( game, c, types.label ), label.get ( ), why ), why.get ( ) );
	report.same ( scene_text ( game ), before.get ( ), "and what was written puts them back, links and texts included" );
	report.expect ( records_take ( game, types.base.health, world::world_write ( game, a, types.base.health ), "{\"armor\":9}", why ), why.get ( ) );
	report.same ( records_json ( game, types.base.health, world::world_read ( game, a, types.base.health ) ), "{\"alive\":true,\"amount\":1.5,\"armor\":9}", "fields that are left out keep their values" );

}

void tests::records_keep_what_json_cannot_hold ( check& report ) {

	world::world game;
	world::type_record made;
	int32_t type = TYPES_NONE;
	stock::text why;
	uint8_t cell [ 40 ] = { };
	uint8_t back [ 40 ] = { };
	uint64_t large = ~0ull;
	int64_t low = -9223372036854775807ll - 1;
	double endless = -1.0 / 0.0;
	uint32_t shape = 1;

	world::world_start ( game );
	made.name = stock::text ( "edge" );
	made.size = 40;
	made.align = 8;
	made.fields.push ( world::field_make ( "large", world::field_kind::UINT64, 0 ) );
	made.fields.push ( world::field_make ( "low", world::field_kind::INT64, 8 ) );
	made.fields.push ( world::field_make ( "endless", world::field_kind::FLOAT64, 16 ) );
	made.fields.push ( world::field_make ( "shape", world::field_kind::UINT32, 24 ) );
	made.fields.push ( world::field_make ( "tiny", world::field_kind::INT8, 28 ) );
	made.fields.push ( world::field_make ( "single", world::field_kind::FLOAT32, 32 ) );
	made.fields [ 3 ].names.push ( stock::text ( "box" ) );
	made.fields [ 3 ].names.push ( stock::text ( "sphere" ) );
	made.fields [ 4 ].was = stock::text ( "small" );

	if ( !report.expect ( world::types_add ( game.types, made, type, why ), why.get ( ) ) )
		return;

	stock::bytes_copy ( cell, &large, 8 );
	stock::bytes_copy ( cell + 8, &low, 8 );
	stock::bytes_copy ( cell + 16, &endless, 8 );
	stock::bytes_copy ( cell + 24, &shape, 4 );
	cell [ 28 ] = 0x80;

	stock::text written = records_json ( game, type, cell );

	report.same ( written, "{\"large\":\"18446744073709551615\",\"low\":\"-9223372036854775808\",\"endless\":\"-inf\",\"shape\":\"sphere\",\"tiny\":-128,\"single\":0.0}", "whole numbers other readers would round go as text, and choices by name" );
	report.expect ( records_take ( game, type, back, written.get ( ), why ), why.get ( ) );
	report.expect ( stock::bytes_equal ( cell, back, 40 ), "and every bit comes back" );
	report.expect ( records_take ( game, type, back, "{\"shape\":0,\"small\":5}", why ) && back [ 24 ] == 0 && back [ 28 ] == 5, "a choice may be given by number, and a field by the name it had before" );
	report.expect ( !records_take ( game, type, back, "{\"shape\":\"cone\"}", why ), "a name that is not a choice is refused" );
	report.same ( why, "edge.shape: it is not one of the field's names", "saying where" );
	report.expect ( !records_take ( game, type, back, "{\"tiny\":-129}", why ) && !records_take ( game, type, back, "{\"tiny\":128}", why ) && !records_take ( game, type, back, "{\"large\":-1}", why ) && !records_take ( game, type, back, "{\"low\":\"9223372036854775808\"}", why ) && !records_take ( game, type, back, "{\"single\":1e39}", why ), "numbers past a field's reach are refused, not wrapped" );

}

void tests::records_refuse_what_does_not_fit ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );
	stock::text why;

	scene_test_fill ( game, types );

	world::entity a = world::entities_at ( game.entities, 0 );
	world::entity b = world::entities_at ( game.entities, 1 );
	world::entity c = world::entities_at ( game.entities, 2 );
	stock::text before = scene_text ( game );
	uint8_t* health = world::world_write ( game, a, types.base.health );
	uint8_t* aim = world::world_write ( game, a, types.aim );

	report.expect ( !records_take ( game, types.base.health, health, "{\"amount\":7,\"armor\":-1}", why ), "a negative number for a natural field" );
	report.same ( why, "health.armor: the number does not fit the field", "is named with its field" );
	report.expect ( !records_take ( game, types.base.health, health, "{\"amount\":7,\"armour\":1}", why ), "a misspelled field" );
	report.same ( why, "health.armour: there is no such field", "is named too" );
	report.expect ( !records_take ( game, types.base.spot, world::world_write ( game, b, types.base.spot ), "{\"floor\":1,\"where\":{\"x\":2,\"y\":\"up\"}}", why ), "text for a number inside a vector" );
	report.same ( why, "spot.where.y: a number is expected", "is found at its depth" );
	report.expect ( !records_take ( game, types.aim, aim, "{\"steps\":[1,2.5,3]}", why ), "a fraction for a whole number" );
	report.same ( why, "aim.steps[1]: a whole number is expected", "is found in its list" );
	report.expect ( !records_take ( game, types.aim, aim, "{\"steps\":[1,2]}", why ), "a list that is too short" );
	report.same ( why, "aim.steps: a list of 3 values is expected", "says how many it takes" );
	report.expect ( !records_take ( game, types.aim, aim, "{\"target\":77}", why ), "a link to nobody" );
	report.same ( why, "aim.target: no entity has that id", "is refused" );
	report.expect ( !records_take ( game, types.label, world::world_write ( game, c, types.label ), "{\"name\":\"new\",\"blob\":\"xyz\"}", why ) && !records_take ( game, types.label, world::world_write ( game, c, types.label ), "{\"name\":\"a\\u0000b\"}", why ), "so are letters that are not hex, and text with a zero in it" );
	report.expect ( !records_take ( game, types.base.health, health, "[1]", why ), "a list is not a component" );
	report.same ( why, "health: an object is expected", "and is refused whole" );
	report.same ( scene_text ( game ), before.get ( ), "nothing is changed by any of them, not even the fields that were fine" );
	report.expect ( records_take ( game, types.base.health, health, "{\"armor\":4,\"color\":\"red\"}", why, true ) && health [ 8 ] == 4, "fields it does not know are passed over when asked" );

}

void tests::records_round_trip_every_built_in_type ( check& report ) {

	world::world game;
	int32_t seen = 0;

	world::world_start ( game );

	for ( int32_t type = 0; type < game.types.types.count ( ); type++ ) {

		const world::type_record& record = game.types.types [ type ];

		if ( record.size == 0 || record.holds_handles )
			continue;

		stock::list < uint8_t > cell;
		stock::list < uint8_t > back;
		stock::text why;

		cell.resize ( record.size );
		back.resize ( record.size );
		stock::bytes_zero ( cell.data ( ), record.size );
		stock::bytes_zero ( back.data ( ), record.size );

		if ( record.defaults.count ( ) == record.size )
			stock::bytes_copy ( cell.data ( ), record.defaults.data ( ), record.size );

		stock::text written = records_json ( game, type, cell.data ( ) );

		seen++;

		if ( !report.expect ( records_take ( game, type, back.data ( ), written.get ( ), why ), why.get ( ) ) )
			continue;

		report.same ( records_json ( game, type, back.data ( ) ), written.get ( ), record.name.get ( ) );

	}

	report.expect ( seen > 40, "every plain built-in type is written and read back" );

}

void tests::records_fill_components_through_actions ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	uint64_t made = workshop::journal_create ( bench.doc );
	stock::text bare = journal_text ( bench );
	stock::text id ( stock::writer ( ).letter ( '@' ).natural ( made ).take ( ) );
	stock::text fill ( stock::writer ( ).add ( "component_fill id=" ).add ( id ).add ( " type=health json=\"{\\\"amount\\\":4.5,\\\"armor\\\":2}\"" ).take ( ) );
	stock::text wrong ( stock::writer ( ).add ( "component_fill id=" ).add ( id ).add ( " type=health json=\"{\\\"amount\\\":1,\\\"armor\\\":-2}\"" ).take ( ) );
	stock::text read ( stock::writer ( ).add ( "component_json id=" ).add ( id ).add ( " type=health" ).take ( ) );

	workshop::action_result refused = workshop::actions_command ( registry, at, wrong.get ( ) );

	report.expect ( !refused.fine && journal_text ( bench ) == bare, "values that do not fit leave the entity without the component" );
	report.same ( refused.message, "health.armor: the number does not fit the field", "and the answer says which one" );

	workshop::action_result filled = workshop::actions_command ( registry, at, fill.get ( ) );

	report.expect ( filled.fine, filled.message.get ( ) );

	workshop::action_result said = workshop::actions_command ( registry, at, read.get ( ) );

	report.same ( said.value, "{\"alive\":false,\"amount\":4.5,\"armor\":2}", "a component is added and filled in one action, and read back as JSON" );

	stock::text full = journal_text ( bench );

	report.expect ( !workshop::actions_command ( registry, at, wrong.get ( ) ).fine && journal_text ( bench ) == full, "a refused fill changes nothing" );
	report.expect ( workshop::journal_undo ( bench.doc ) && journal_text ( bench ) == bare && workshop::journal_redo ( bench.doc ) && journal_text ( bench ) == full, "the fill is one undo step" );

}

void tests::records_tests ( suite& into ) {

	into.add ( "records_write_components_as_json", records_write_components_as_json );
	into.add ( "records_come_back_the_same", records_come_back_the_same );
	into.add ( "records_keep_what_json_cannot_hold", records_keep_what_json_cannot_hold );
	into.add ( "records_refuse_what_does_not_fit", records_refuse_what_does_not_fit );
	into.add ( "records_round_trip_every_built_in_type", records_round_trip_every_built_in_type );
	into.add ( "records_fill_components_through_actions", records_fill_components_through_actions );

}