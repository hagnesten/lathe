#include "tests/meeting_tests/meeting_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "play/meeting/meeting.h"
#include "workshop/configuring/configuring.h"
#include "workshop/project/project.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

void tests::meeting_rules_read_write_and_refuse ( check& report ) {

	play::meeting_rules rules;
	stock::lines_writer written;
	stock::lines_document document;
	play::meeting_rules back;
	stock::text why;

	report.expect ( play::meeting_plain ( rules ), "nothing is named or parted at first" );
	report.expect ( play::meeting_name ( rules, 3, stock::text ( "bullets" ), why ), "a layer takes a name" );
	report.expect ( !play::meeting_name ( rules, 4, stock::text ( "bullets" ), why ), "which no other layer may have" );
	report.expect ( !play::meeting_name ( rules, 4, stock::text ( "12" ), why ), "nor may a name be a number" );
	play::meeting_part ( rules, 3, 3, true );
	play::meeting_part ( rules, 9, 3, true );
	play::meeting_write ( rules, written );
	report.expect ( stock::text ( written.out.get ( ), written.out.size ( ) ) == "layer 3 \"bullets\" apart 3 9\n", "each pair is written once" );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::meeting_read ( document, 0, back, why ), "and read again" );
	report.expect ( back.names [ 3 ] == "bullets" && back.apart [ 3 ] == 0x208u && back.apart [ 9 ] == 0x8u, "for both layers" );
	report.same ( play::meeting_find ( back, stock::text ( "bullets" ) ), 3, "found by name" );
	report.same ( play::meeting_find ( back, stock::text ( "31" ) ), 31, "or by number" );
	report.same ( play::meeting_find ( back, stock::text ( "32" ) ), MEETING_NONE, "of which there are 32" );

	const char* wrong [ 4 ] = { "layer 32 \"far\"\n", "layer 1 far\n", "layer 1 \"far\" apart\n", "layer 1 \"far\" apart 40\n" };

	for ( const char* one : wrong )
		report.expect ( stock::lines_read ( one, stock::length ( one ), document ) && !play::meeting_read ( document, 0, back, why ), one );

}

void tests::meeting_parted_layers_pass_and_wake_what_slept ( check& report ) {

	bodies_bench bench;
	play::meeting_rules rules;

	bodies_bench_start ( bench );

	world::entity floor = surfaces_slab ( bench.game, 0.0, 0.0, 0.0, 10.0f, 1.0f, 10.0f );
	world::entity crate = bodies_solid ( bench.game, 0.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );
	uint32_t layer = 5;

	stock::bytes_copy ( world::world_write ( bench.game, floor, bench.game.types.collider_3d ) + __builtin_offsetof ( lathe::collider_3d, layer ), &layer, 4 );
	bodies_run ( bench, 180 );
	report.close ( bodies_where ( bench.game, crate ).y, 1.0, 0.01, "the crate rests on the floor" );
	play::meeting_part ( rules, 0, 5, true );
	play::meeting_apply ( rules, bench.game );
	bodies_run ( bench, 60 );
	report.close ( bodies_where ( bench.game, crate ).y, 1.0 - 9.81 * 0.5, 0.1, "and falls through it for a second once their layers part, though it slept" );

}

void tests::meeting_actions_change_the_project ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "meeting", root ) == os::file_error::NONE, "a folder for the project is made" ) )
		return;

	stock::text file = stock::path_join ( root, stock::text ( "Kite.project" ) );
	workshop::project game;
	workshop::project back;
	stock::lines_writer written;
	workshop::action_context at;
	workshop::action_values named;
	workshop::action_values parted;
	workshop::action_result out;
	stock::text why;

	game.file = file;
	game.name = stock::text ( "Kite" );
	game.scene = stock::text ( "Kite.scene" );
	game.module = stock::text ( "module" );
	workshop::project_write ( game, written );
	os::file_save ( file, written.out.get ( ), written.out.size ( ) );
	at.game = &game;
	named.names.push ( stock::text ( "layer" ) );
	named.values.push ( stock::text ( "7" ) );
	named.names.push ( stock::text ( "name" ) );
	named.values.push ( stock::text ( "ghosts" ) );
	parted.names.push ( stock::text ( "a" ) );
	parted.values.push ( stock::text ( "ghosts" ) );
	parted.names.push ( stock::text ( "b" ) );
	parted.values.push ( stock::text ( "0" ) );
	parted.names.push ( stock::text ( "on" ) );
	parted.values.push ( stock::text ( "off" ) );
	report.expect ( !workshop::configuring_layer_touch ( at, parted, out ), "a layer no one named is refused" );
	report.expect ( workshop::configuring_layer_name ( at, named, out ) && workshop::configuring_layer_touch ( at, parted, out ), "a layer is named, then parted from another by that name" );
	report.expect ( out.message == "ghosts and Layer 0 pass through each other", out.message.get ( ) );
	report.expect ( workshop::project_open ( file, back, why ) && back.layers.names [ 7 ] == "ghosts" && back.layers.apart [ 0 ] == 0x80u, "and the project file keeps both" );
	os::folder_remove_tree ( root );

}

void tests::meeting_tests ( suite& into ) {

	into.add ( "meeting_rules_read_write_and_refuse", meeting_rules_read_write_and_refuse );
	into.add ( "meeting_parted_layers_pass_and_wake_what_slept", meeting_parted_layers_pass_and_wake_what_slept );
	into.add ( "meeting_actions_change_the_project", meeting_actions_change_the_project );

}