#include "tests/enlisting_tests/enlisting_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "input/maps/maps.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "program/editing/editing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/enlisting/enlisting.h"
#include "workshop/strolling/strolling.h"
#include "world/scenes/scenes.h"

bool tests::enlisting_waits ( program::doing_state& state, workshop::shell& made, code::live_watch& watch ) {

	for ( int32_t i = 0; i < 400 && !made.player_wanted.empty ( ); i++ ) {

		program::editing_swap ( state, made, watch );
		os::clock_rest ( 50000000ll );

	}

	if ( !made.player_wanted.empty ( ) && !made.errors.problems.items.empty ( ) )
		made.status = stock::writer ( ).add ( made.errors.problems.items [ 0 ].file ).add ( ": " ).add ( made.errors.problems.items [ 0 ].message ).take ( );

	return made.player_wanted.empty ( );

}

bool tests::enlisting_file_holds ( const stock::text& path, const char* words ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ).find ( words ) >= 0;

}

double tests::enlisting_depth ( const play::play_state& play, uint64_t id ) {

	world::entity one = world::scenes_find ( *play.in, id );
	double found = -1000.0;

	if ( one.valid ( ) && world::world_has ( *play.in, one, play.in->types.position ) )
		stock::bytes_copy ( &found, world::world_read ( *play.in, one, play.in->types.position ) + 16, 8 );

	return found;

}

void tests::enlisting_controls_take_free_numbers ( check& report ) {

	const char* words = "lathe actions 1\naction fire button 0\naction walk stick move\naction jump button 5\n";
	const char* clash = "lathe actions 1\naction jump stick move\n";
	workshop::bindings_edit edit;
	workshop::bindings_edit other;
	stock::text why;
	stock::text parts ( workshop::strolling_kit.parts );
	stock::text kept = parts;

	report.expect ( input::maps_read ( words, stock::length ( words ), edit.made, why ), why.get ( ) );
	report.expect ( workshop::enlisting_controls ( edit, workshop::strolling_kit, parts, why ), why.get ( ) );
	report.expect ( input::actions_find ( edit.made, "move" ) == ACTIONS_NONE && input::actions_find ( edit.made, "look" ) != ACTIONS_NONE, "a stick that moves already is used, and the missing one is added" );
	report.expect ( parts.find ( "JUMP = 32," ) >= 0 && parts.find ( "CROUCH = 2," ) >= 0 && parts.find ( "SPRINT = 4\n" ) >= 0, "the code uses the project's number for jump and free ones for the rest" );
	report.same ( edit.made.actions.count ( ), 6, "nothing is added twice" );
	report.expect ( input::maps_read ( clash, stock::length ( clash ), other.made, why ) && !workshop::enlisting_controls ( other, workshop::strolling_kit, kept, why ) && why.find ( "jump" ) >= 0, "an action that means something else is named" );

}

void tests::enlisting_adds_a_player_to_a_project ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "enlisting_adds_a_player_to_a_project", tools, sdk, root ) )
		return;

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/EnlistingTest" );
	stock::text folder = stock::path_join ( root, "EnlistingTest/module/first_person" );

	report.expect ( workshop::starter_make ( root, stock::text ( "EnlistingTest" ), path, why ), why.get ( ) );

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		fonts::face font;
		code::live_watch watch;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		made->hub = true;
		made->hub_choice = path;

		if ( report.expect ( program::editing_open_choice ( state, *made ) && program::editing_watch ( state, watch ), made->status.get ( ) ) ) {

			workshop::shell_act ( *made, "input_action_add name=fire" );

			int32_t before = world::scenes_count ( *state.game, state.scene );

			workshop::shell_act ( *made, "player_add kind=first_person" );
			report.expect ( made->player_wanted == "first_person", made->status.get ( ) );
			report.expect ( enlisting_file_holds ( stock::path_join ( folder, "parts/parts.h" ), "JUMP = 2," ), "its code uses the numbers the project had free" );
			report.expect ( enlisting_file_holds ( stock::path_join ( folder, "rules/rules.cpp" ), "void first_person::first_person_walk" ), "and has a namespace and system names of its own" );

			bool added = enlisting_waits ( state, *made, watch );

			report.expect ( added, made->status.get ( ) );
			report.expect ( made->status.find ( "added the player" ) >= 0, made->status.get ( ) );
			report.same ( world::scenes_count ( *state.game, state.scene ), before + 2, "the player and its eyes are in the scene once the code is built" );

			uint64_t id = made->at->selection.empty ( ) ? 0 : made->at->selection [ 0 ];

			workshop::shell_act ( *made, "play_start" );
			workshop::shell_play_ticks ( *made, 10 );

			double began = enlisting_depth ( made->play, id );

			play::play_hold_action ( made->play, "move", 30, 0.0f, -1.0f, why );
			workshop::shell_play_ticks ( *made, 30 );
			report.expect ( began - enlisting_depth ( made->play, id ) > 1.0, "it walks when the project plays" );
			workshop::shell_play ( *made, false );

			workshop::shell_act ( *made, "player_add kind=first_person" );
			report.same ( world::scenes_count ( *state.game, state.scene ), before + 4, "a second one needs no build" );
			workshop::shell_act ( *made, "edit_undo" );
			workshop::shell_act ( *made, "edit_undo" );
			report.same ( world::scenes_count ( *state.game, state.scene ), before, "undo takes the players away" );
			workshop::shell_act ( *made, "edit_undo" );
			report.expect ( !os::file_exists ( stock::path_join ( folder, "rules/rules.cpp" ) ), "and then the code and the controls" );

		}

		code::watch_stop ( watch );
		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::enlisting_places_every_kind ( check& report ) {

	const char* kinds [ ] = { "third_person", "driving", "platformer", "top_down" };
	const int32_t sizes [ ] = { 6, 15, 3, 2 };
	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text path;
	stock::text why;

	if ( !driver_prepare ( "enlisting_places_every_kind", tools, sdk, root ) )
		return;

	stock::text objects = stock::path_join ( stock::path_parent ( stock::path_parent ( sdk ) ), "build/modules/EnlistingKinds" );

	report.expect ( workshop::starter_make ( root, stock::text ( "EnlistingKinds" ), path, why ), why.get ( ) );

	{

		program::doing_state state;
		stock::list < uint8_t > bytes;
		fonts::face font;
		code::live_watch watch;
		workshop::shell* made = stock::create < workshop::shell > ( stock::memory_tag::TESTS );

		fonts::pixel_font_open ( bytes, font );
		workshop::shell_start ( *made, nullptr, state.registry, state.at, &font, true );
		made->hub = true;
		made->hub_choice = path;

		if ( report.expect ( program::editing_open_choice ( state, *made ) && program::editing_watch ( state, watch ), made->status.get ( ) ) ) {

			int32_t before = world::scenes_count ( *state.game, state.scene );

			for ( const char* kind : kinds )
				workshop::shell_act ( *made, workshop::action_line ( "player_add" ).text ( "kind", stock::text ( kind ) ) );

			bool added = enlisting_waits ( state, *made, watch );

			report.expect ( added, made->status.get ( ) );
			workshop::shell_act ( *made, "edit_undo" );
			report.same ( world::scenes_count ( *state.game, state.scene ), before, "one build brings the code of them all" );

			for ( int32_t i = 0; i < 4; i++ ) {

				workshop::action_result placed = workshop::shell_act ( *made, stock::writer ( ).add ( "player_place kind=" ).add ( kinds [ i ] ).get ( ) );

				report.expect ( placed.fine, placed.message.get ( ) );
				before += sizes [ i ];
				report.same ( world::scenes_count ( *state.game, state.scene ), before, kinds [ i ] );

			}

			workshop::shell_act ( *made, "play_start" );
			workshop::shell_play_ticks ( *made, 60 );
			report.expect ( made->play.playing && made->play.ticks == 60, "all of them play together" );
			workshop::shell_play ( *made, false );

		}

		code::watch_stop ( watch );
		stock::destroy ( made );
		program::doing_close ( state );

	}

	if ( os::file_is_folder ( objects ) )
		os::folder_remove_tree ( objects );

	os::folder_remove_tree ( root );

}

void tests::enlisting_tests ( suite& into ) {

	into.add ( "enlisting_controls_take_free_numbers", enlisting_controls_take_free_numbers );
	into.add ( "enlisting_adds_a_player_to_a_project", enlisting_adds_a_player_to_a_project );
	into.add ( "enlisting_places_every_kind", enlisting_places_every_kind );

}