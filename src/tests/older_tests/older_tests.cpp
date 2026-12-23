#include "tests/older_tests/older_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/live_tests/live_tests.h"
#include "code/reflect/emit/emit.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/random/random.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "workshop/retaining/retaining.h"
#include "world/binary/binary.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"

int32_t tests::older_type ( world::world& into, const char* name, world::type_role role, int32_t size, const stock::list < world::field_record >& fields ) {

	world::type_record made;
	stock::text why;
	int32_t id = TYPES_NONE;

	made.name = stock::text ( name );
	made.role = role;
	made.size = size;
	made.align = 4;
	made.fields = fields;
	world::types_add ( into.types, stock::move ( made ), id, why );

	return id;

}

stock::text tests::older_words ( const world::world& in, uint32_t scene ) {

	stock::lines_writer out;

	world::scenes_save ( in, scene, out );

	return out.out.take ( );

}

double tests::older_value ( const world::world& in, world::entity one, const char* path ) {

	stock::text whole ( path );
	int32_t dot = whole.find ( "." );
	int32_t type = world::types_find ( in.types, whole.part ( 0, dot ).get ( ) );
	const world::type_record* record = world::types_at ( in.types, type );
	const world::field_record* field = record ? world::types_field ( *record, whole.part ( dot + 1, whole.size ( ) - dot - 1 ).get ( ) ) : nullptr;
	const uint8_t* cell = field ? world::world_read ( in, one, type ) : nullptr;

	return cell ? world::binary_number ( cell + field->offset, field->kind == world::field_kind::RECORD ? world::field_kind::INT32 : field->kind ) : -12345.0;

}

void tests::older_mend_foe ( const lathe::older& from, void* now ) {

	float seconds = static_cast < float > ( from.number ( "delay_ms", 250.0 ) / 1000.0 + from.version );

	if ( !from.has ( "nothing" ) && from.number ( "nothing", 7.0 ) == 7.0 )
		stock::bytes_copy ( static_cast < uint8_t* > ( now ) + 4, &seconds, 4 );

}

void tests::older_mend_stats ( const lathe::older& from, void* now ) {

	int32_t sum = static_cast < int32_t > ( from.number ( "armor" ) + from.number ( "health" ) );

	stock::bytes_copy ( now, &sum, 4 );

}

void tests::older_start ( world::world& into, int32_t age ) {

	stock::list < world::field_record > stats;
	stock::list < world::field_record > foe;

	world::world_start ( into );

	if ( age == 0 )
		return;

	stats.push ( world::field_make ( age == 1 ? "health" : "total", world::field_kind::INT32, 0 ) );
	stats.push ( world::field_make ( age == 1 ? "armor" : "luck", world::field_kind::INT32, 4 ) );

	int32_t inner = older_type ( into, "game::stats", world::type_role::VALUE, 8, stats );

	foe.push ( world::field_make ( "speed", age == 1 ? world::field_kind::FLOAT32 : world::field_kind::INT32, 0 ) );
	foe.push ( world::field_make ( age == 1 ? "delay_ms" : "delay", world::field_kind::FLOAT32, 4 ) );
	foe.push ( world::field_make ( "base", world::field_kind::RECORD, 8, 1, inner ) );
	foe.push ( world::field_make ( "steps", world::field_kind::INT32, 16, age == 1 ? 3 : 2 ) );

	int32_t outer = older_type ( into, "game::foe", world::type_role::COMPONENT, age == 1 ? 28 : 24, foe );

	if ( age < 3 )
		return;

	into.types.types [ inner ].version = 2;
	into.types.types [ inner ].upgrade = older_mend_stats;
	into.types.types [ outer ].version = 3;
	into.types.types [ outer ].upgrade = older_mend_foe;

}

void tests::older_values_without_code_stay_in_the_scene ( check& report ) {

	world::world game;
	world::scene_set set;
	stock::text why;
	const char* scene =
		"lathe scene 1\n"
		"@4 entity\n"
		"@4 name.value \"door\"\n"
		"@4 game::foe.speed 2.5\n"
		"@4 game::foe.target @4\n"
		"@4 game::foe.title \"the \\\"third\\\" one\"\n"
		"@4 game::marked\n";

	older_start ( game, 0 );
	world::scenes_start ( set, 1 );

	uint32_t level = world::scenes_load ( game, set, "level", scene, stock::length ( scene ), why );

	report.expect ( level != SCENE_NONE && world::leftovers_count ( game ) == 4, why.empty ( ) ? "a scene opens without the code of its components" : why.get ( ) );
	report.same ( older_words ( game, level ).get ( ), scene, "and saves with every value it had" );

	stock::list < world::field_record > fields;

	fields.push ( world::field_make ( "speed", world::field_kind::FLOAT32, 0 ) );
	older_type ( game, "game::foe", world::type_role::COMPONENT, 4, fields );
	world::leftovers_settle ( game );

	world::entity door = world::scenes_find ( game, 4 );

	report.expect ( older_value ( game, door, "game::foe.speed" ) == 2.5 && world::leftovers_count ( game ) == 3, "code that comes back finds its value, and the rest stays" );
	world::world_destroy ( game, door );
	report.same ( world::leftovers_count ( game ), 0, "values go with their entity" );

	const char* wrong = "lathe scene 1\n@5 entity\n@5 position.nothing 1\n";

	report.expect ( world::scenes_load ( game, set, "wrong", wrong, stock::length ( wrong ), why ) == SCENE_NONE && why.find ( "line 3" ) >= 0, "a field that an engine component does not have is still refused with its line" );

}

void tests::older_fields_change_kind_name_and_length ( check& report ) {

	world::world game;
	world::scene_set set;
	stock::text why;
	stock::list < world::field_record > fields;
	const char* scene = "lathe scene 1\n@4 entity\n@4 game::enemy.pace 2.6\n@4 game::enemy.alive 1\n@4 game::enemy.level 70000\n@4 game::enemy.slots 1 2 3\n@4 game::enemy.share true\n@4 game::enemy.words \"abc\"\n";

	older_start ( game, 0 );
	fields.push ( world::field_make ( "speed", world::field_kind::INT32, 0 ) );
	fields.back ( ).was = stock::text ( "pace" );
	fields.push ( world::field_make ( "alive", world::field_kind::BOOLEAN, 4 ) );
	fields.push ( world::field_make ( "level", world::field_kind::UINT16, 6 ) );
	fields.push ( world::field_make ( "slots", world::field_kind::INT32, 8, 2 ) );
	fields.back ( ).was = stock::text ( "places" );
	fields.push ( world::field_make ( "share", world::field_kind::FLOAT32, 16 ) );
	fields.push ( world::field_make ( "words", world::field_kind::INT32, 20 ) );

	int32_t type = older_type ( game, "game::foe", world::type_role::COMPONENT, 24, fields );

	game.types.types [ type ].was = stock::text ( "game::enemy" );
	world::scenes_start ( set, 1 );

	uint32_t level = world::scenes_load ( game, set, "level", scene, stock::length ( scene ), why );
	world::entity one = world::scenes_find ( game, 4 );

	report.expect ( level != SCENE_NONE && world::world_has ( game, one, type ), why.empty ( ) ? "a component with a new name takes the values of its old one" : why.get ( ) );
	report.expect ( older_value ( game, one, "game::foe.speed" ) == 3.0 && older_value ( game, one, "game::foe.alive" ) == 1.0 && older_value ( game, one, "game::foe.level" ) == 65535.0 && older_value ( game, one, "game::foe.share" ) == 1.0, "numbers are rounded and held to what their new kind can hold" );
	report.expect ( older_value ( game, one, "game::foe.slots" ) == 1.0 && older_words ( game, level ).find ( "@4 game::foe.words \"abc\"\n" ) >= 0, "a shorter row keeps its start, and words where a number is wanted are kept aside" );
	report.expect ( world::scene_set_line ( game, level, "@4 game::foe.places.1 8\n", 24, why ) && older_value ( game, one, "game::foe.slots" ) == 1.0 && older_words ( game, level ).find ( "@4 game::foe.slots 1 8\n" ) >= 0, "one part of a row is found by the name the row had before" );
	report.expect ( !world::scene_set_line ( game, level, "@4 game::foe.speed 2.5\n", 23, why ) && why.find ( "whole number" ) >= 0, "a value typed by hand is still held to its kind" );

}

void tests::older_records_are_read_by_their_shape ( check& report ) {

	world::world before;
	world::world after;
	world::scene_set set;
	stock::text why;
	const char* scene = "lathe scene 1\n@4 entity\n@4 game::foe.speed 2\n@4 game::foe.delay_ms 500\n@4 game::foe.base 10 20\n@4 game::foe.steps 7 8 9\n";

	older_start ( before, 1 );
	world::scenes_start ( set, 1 );

	stock::text words = older_words ( before, world::scenes_load ( before, set, "level", scene, stock::length ( scene ), why ) );

	report.expect ( words.find ( "\nshape game::stats 1 health 1 armor 1\n" ) > 0, words.get ( ) );
	world::world_start ( after );

	stock::list < world::field_record > stats;
	stock::list < world::field_record > foe;

	stats.push ( world::field_make ( "luck", world::field_kind::INT32, 0 ) );
	stats.push ( world::field_make ( "armor", world::field_kind::INT32, 4 ) );
	stats.push ( world::field_make ( "life", world::field_kind::INT32, 8 ) );
	stats.back ( ).was = stock::text ( "health" );
	foe.push ( world::field_make ( "base", world::field_kind::RECORD, 0, 1, older_type ( after, "game::stats", world::type_role::VALUE, 12, stats ) ) );

	int32_t type = older_type ( after, "game::foe", world::type_role::COMPONENT, 12, foe );
	int32_t read [ 3 ] = { };

	world::scenes_start ( set, 1 );

	bool fine = world::scenes_load ( after, set, "level", words.get ( ), words.size ( ), why ) != SCENE_NONE;
	const uint8_t* cell = world::world_read ( after, world::scenes_find ( after, 4 ), type );

	if ( report.expect ( fine && cell, why.empty ( ) ? "the scene opens with the record's new fields" : why.get ( ) ) )
		stock::bytes_copy ( read, cell, 12 );

	report.expect ( read [ 0 ] == 0 && read [ 1 ] == 20 && read [ 2 ] == 10, "each value goes to the field of its name" );

}

void tests::older_upgrades_run_once_from_text_and_binary ( check& report ) {

	world::world before;
	world::world after;
	world::scene_set set;
	stock::text why;
	stock::list < uint8_t > bytes;
	const char* scene = "lathe scene 1\n@4 entity\n@4 game::foe.speed 2\n@4 game::foe.delay_ms 500\n@4 game::foe.base 10 20\n@4 game::foe.steps 7 8 9\n";

	older_start ( before, 1 );
	world::scenes_start ( set, 1 );

	stock::text words = older_words ( before, world::scenes_load ( before, set, "level", scene, stock::length ( scene ), why ) );

	world::binary_write ( before, bytes );

	for ( int32_t way = 0; way < 2; way++ ) {

		older_start ( after, 3 );
		world::scenes_start ( set, 1 );

		uint32_t level = way == 0 ? world::scenes_load ( after, set, "level", words.get ( ), words.size ( ), why ) : world::binary_read ( after, bytes.data ( ), bytes.count ( ), why ) ? 1 : SCENE_NONE;
		world::entity one = world::scenes_find ( after, 4 );
		const char* kind = way == 0 ? "a scene file" : "a snapshot";

		report.expect ( level != SCENE_NONE && older_value ( after, one, "game::foe.delay" ) == 1.5, stock::writer ( ).add ( kind ).add ( " runs the upgrade with the old value and version" ).take ( ).get ( ) );
		report.expect ( older_value ( after, one, "game::foe.speed" ) == 2.0 && older_value ( after, one, "game::foe.base" ) == 30.0, stock::writer ( ).add ( kind ).add ( " upgrades the record inside as well" ).take ( ).get ( ) );
		report.same ( world::leftovers_count ( after ), 0, "values an upgrade has seen are not kept aside" );

		if ( way > 0 )
			continue;

		stock::text now = older_words ( after, level );
		world::world again;
		world::scene_set other;

		older_start ( again, 3 );
		world::scenes_start ( other, 1 );
		report.expect ( now.find ( "\nshape game::foe 3\n" ) > 0 && now.find ( "\nshape game::stats 2 total 1 luck 1\n" ) > 0, now.get ( ) );
		report.expect ( world::scenes_load ( again, other, "level", now.get ( ), now.size ( ), why ) != SCENE_NONE && older_value ( again, world::scenes_find ( again, 4 ), "game::foe.delay" ) == 1.5, "a scene saved since is not upgraded again" );
		report.same ( older_words ( again, 1 ).get ( ), now.get ( ), "and stays the same, letter for letter" );

	}

}

void tests::older_values_undo_with_their_entity ( check& report ) {

	world::world game;
	world::scene_set set;
	workshop::document doc;
	stock::text why;
	const char* scene = "lathe scene 1\n@4 entity\n@4 game::foe.speed 2\n@4 game::other\n@5 entity\n@5 game::foe.speed 3\n";

	older_start ( game, 0 );
	world::scenes_start ( set, 1 );

	uint32_t level = world::scenes_load ( game, set, "level", scene, stock::length ( scene ), why );

	workshop::journal_open ( doc, "level", game, set, level );
	report.expect ( workshop::journal_destroy ( doc, 4 ) && world::leftovers_count ( game ) == 1 && workshop::journal_undo ( doc ) && world::leftovers_count ( game ) == 3, "an entity that comes back brings its kept values" );
	report.same ( older_words ( game, level ).get ( ), scene, "in the same order" );
	workshop::retaining_drop_from ( doc, 4, "game::foe" );
	report.same ( world::leftovers_count ( game ), 2, "the values of one component are dropped" );
	workshop::retaining_drop_from ( doc, 4, nullptr );
	report.same ( world::leftovers_count ( game ), 1, "or all of an entity's" );
	report.expect ( workshop::journal_undo ( doc ) && workshop::journal_undo ( doc ), "both steps undo" );
	report.same ( older_words ( game, level ).get ( ), scene, "and the scene is as it was" );
	report.expect ( workshop::journal_redo ( doc ) && world::leftovers_count ( game ) == 2, "redo drops them again" );

}

void tests::older_code_comes_and_goes_while_it_runs ( check& report ) {

	world::world game;
	world::schedule plan;
	code::live_session live;
	live_bench bench;

	if ( !live_begin ( "older_code_comes_and_goes", bench, game, plan, live, report ) )
		return;

	world::scene_set set;
	code::build_result made;
	stock::text why;
	bool swapped = false;
	const char* scene = "lathe scene 1\n@4 entity\n@4 game::mover.speed 6\n";
	const char* gone = "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::resource]] score { int64_t points = 0; };\n}\n";
	const char* back = "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component, lathe::was ( mover ), lathe::version ( 2 )]] walker { float doubled = 1; };\nstruct [[lathe::resource]] score { int64_t points = 0; };\n}\n";
	const char* again = "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::component, lathe::version ( 3 )]] walker { float tripled = 1; };\nstruct [[lathe::resource]] score { int64_t points = 0; };\n}\n";

	world::scenes_start ( set, 1 );

	uint32_t level = world::scenes_load ( game, set, "level", scene, stock::length ( scene ), why );

	live_write ( bench, "game/game.h", gone );
	live_write ( bench, "game/game.cpp", "#include \"game.h\"\n" );
	report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && swapped, live.problem.empty ( ) ? "code without the component is swapped in" : live.problem.get ( ) );
	report.expect ( older_words ( game, level ).find ( "@4 game::mover.speed 6.0\n" ) > 0, older_words ( game, level ).get ( ) );
	live_write ( bench, "game/game.h", back );
	report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && swapped, live.problem.empty ( ) ? "code with the component under a new name is swapped in" : live.problem.get ( ) );
	report.expect ( world::world_has ( game, world::scenes_find ( game, 4 ), world::types_find ( game.types, "game::walker" ) ) && older_words ( game, level ).find ( "@4 game::walker.speed 6.0\n" ) > 0, older_words ( game, level ).get ( ) );
	live_write ( bench, "game/game.h", again );
	live_write ( bench, "game/game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::upgrade]]\nvoid mend ( const lathe::older& from, walker& now ) {\n\tif ( from.version < 3 )\n\t\tnow.tripled = static_cast < float > ( from.number ( \"doubled\", 5 ) * 1.5 );\n}\n}\n" );
	report.expect ( code::live_update ( live, bench.tools, 0, made, swapped ) && swapped, live.problem.empty ( ) ? "code with an upgrade is swapped in" : live.problem.get ( ) );
	report.expect ( older_value ( game, world::scenes_find ( game, 4 ), "game::walker.tripled" ) == 1.5 && older_words ( game, level ).find ( "doubled" ) < 0 && older_words ( game, level ).find ( "@4 game::walker.speed 6.0\n" ) > 0, older_words ( game, level ).get ( ) );
	code::live_stop ( live );
	report.expect ( os::folder_remove_tree ( bench.root ) == os::file_error::NONE, "the test folder is removed" );

}

void tests::older_upgrades_are_read_from_code ( check& report ) {

	auto answers = [ ] ( const char* type, const char* function, const char* wanted ) {

		code::model made;
		code::problems found;
		stock::writer header;
		stock::writer body;
		stock::writer said;

		header.add ( "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct " ).add ( type ).add ( " foe { int32_t health = 1; };\n}\n" );
		body.add ( "#include \"game.h\"\nnamespace game {\n[[lathe::upgrade]]\n" ).add ( function ).add ( " { }\n}\n" );

		bool built = generator_build ( header.get ( ), body.get ( ), made, found );

		code::problems_write ( found, said );

		return *wanted ? !built && stock::text ( said.get ( ), said.size ( ) ).find ( wanted ) >= 0 : built;

	};

	const char* good = "void mend ( const lathe::older& from, foe& now )";

	report.expect ( answers ( "[[lathe::component, lathe::version ( 2 )]]", good, "" ), "an upgrade of a type with a version" );
	report.expect ( answers ( "[[lathe::component]]", good, "no version yet" ), "a type without a version" );
	report.expect ( answers ( "[[lathe::component, lathe::version ( 0 )]]", good, "whole number from 1" ), "a version of 0" );
	report.expect ( answers ( "[[lathe::component, lathe::version ( 2 ), lathe::was]]", good, "the name the type had" ), "a name left out" );
	report.expect ( answers ( "[[lathe::component, lathe::version ( 2 )]]", "void mend ( foe& now )", "takes what was saved" ), "an upgrade without what was saved" );
	report.expect ( answers ( "[[lathe::component, lathe::version ( 2 )]]", "void mend ( const lathe::older& from, lathe::position& now )", "own types" ), "an upgrade of an engine type" );

}

void tests::older_scenes_survive_damage ( check& report ) {

	const char* scene = "lathe scene 1\nshape game::foe 1\nshape game::stats 1 health 1 armor 1\n@4 entity\n@4 game::foe.speed 2\n@4 game::foe.delay_ms 500\n@4 game::foe.base 10 20\n@4 game::foe.steps 7 8 9\n@4 game::lost.value @4 \"x\" 1.5\n";
	int32_t size = stock::length ( scene );
	stock::random_state random = stock::random_seeded ( 293, 1 );
	stock::list < uint8_t > whole;
	world::world before;
	int32_t opened = 0;

	older_start ( before, 1 );

	world::entity one = world::world_create ( before );

	world::world_add ( before, one, world::types_find ( before.types, "game::foe" ) );
	world::binary_write ( before, whole );

	for ( int32_t round = 0; round < 3000; round++ ) {

		world::world game;
		world::scene_set set;
		stock::text why;
		bool text = ( round & 1 ) == 0;
		stock::list < uint8_t > bytes;

		if ( text )
			bytes.add ( reinterpret_cast < const uint8_t* > ( scene ), size );
		else
			bytes = whole;

		for ( int32_t hit = 0; hit < 1 + round % 4; hit++ )
			bytes [ static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( bytes.count ( ) ) ) ] = text ? static_cast < uint8_t > ( " 0123456789@\"\n.-abz" [ stock::random_next ( random ) % 19 ] ) : static_cast < uint8_t > ( stock::random_next ( random ) );

		older_start ( game, 3 );
		world::scenes_start ( set, 1 );

		if ( text )
			opened += world::scenes_load ( game, set, "level", reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) != SCENE_NONE ? 1 : 0;
		else
			opened += world::binary_read ( game, bytes.data ( ), bytes.count ( ), why ) ? 1 : 0;

	}

	report.expect ( opened > 0, "damaged scenes and snapshots are read or refused, never more" );

}

void tests::older_tests ( suite& into ) {

	into.add ( "older_values_without_code_stay_in_the_scene", older_values_without_code_stay_in_the_scene );
	into.add ( "older_fields_change_kind_name_and_length", older_fields_change_kind_name_and_length );
	into.add ( "older_records_are_read_by_their_shape", older_records_are_read_by_their_shape );
	into.add ( "older_upgrades_run_once_from_text_and_binary", older_upgrades_run_once_from_text_and_binary );
	into.add ( "older_values_undo_with_their_entity", older_values_undo_with_their_entity );
	into.add ( "older_code_comes_and_goes_while_it_runs", older_code_comes_and_goes_while_it_runs );
	into.add ( "older_upgrades_are_read_from_code", older_upgrades_are_read_from_code );
	into.add ( "older_scenes_survive_damage", older_scenes_survive_damage );

}