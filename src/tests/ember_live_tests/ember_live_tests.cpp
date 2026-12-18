#include "tests/ember_live_tests/ember_live_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/live/checks/checks.h"
#include "world/snapshots/snapshots.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::ember_live_copy ( const stock::text& from, const stock::text& to ) {

	stock::list < os::folder_entry > found;

	if ( os::folder_walk ( from, found ) != os::file_error::NONE || !code::build_make_folder ( to ) )
		return false;

	for ( const os::folder_entry& entry : found ) {

		stock::text target = stock::path_join ( to, entry.name );

		if ( entry.folder ) {

			if ( !code::build_make_folder ( target ) )
				return false;

			continue;

		}

		if ( os::file_copy ( stock::path_join ( from, entry.name ), target, true ) != os::file_error::NONE )
			return false;

	}

	return true;

}

bool tests::ember_live_ready ( const char* test, stock::text& root, stock::text& modules, stock::text& out ) {

	code::toolset tools;
	code::build_request asked;
	stock::text folder;

	if ( !code::tools_find ( code::tool_places_here ( nullptr ), tools ) ) {

		build_skipped ( test, "clang and lld are not installed" );

		return false;

	}

	if ( !ember::live_request ( asked, folder ) ) {

		build_skipped ( test, "samples/ember/module is not beside this program" );

		return false;

	}

	if ( os::folder_temp_make ( "lathe-ember", root ) != os::file_error::NONE )
		return false;

	modules = stock::path_join ( root, "module" );
	out = stock::path_join ( root, "out" );

	return ember_live_copy ( folder, modules );

}

bool tests::ember_live_swap_text ( const stock::text& path, const char* before, const char* after ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	stock::text whole ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	int32_t at = whole.find ( before );

	if ( at < 0 )
		return false;

	stock::writer made;
	int32_t skip = stock::length ( before );

	made.add ( whole.get ( ), at ).add ( after ).add ( whole.get ( ) + at + skip, whole.size ( ) - at - skip );

	return os::file_save ( path, made.get ( ), made.size ( ) ) == os::file_error::NONE;

}

int32_t tests::ember_live_number ( const ember::live_game& state, const char* field ) {

	int32_t value = -1;

	ember::live_get_field ( *state.in, "ember::arena_state", field, &value, 4 );

	return value;

}

void tests::ember_modules_replay_identically ( check& report ) {

	stock::text root;
	stock::text modules;
	stock::text out;

	if ( !ember_live_ready ( "ember_modules_replay_identically", root, modules, out ) )
		return;

	ember::game_options options;
	stock::text why;

	options.seeded = true;
	options.seed = 7;
	options.pilot = true;
	options.record = "tape";
	options.modules = modules.get ( );
	options.modules_out = out.get ( );

	ember::live_game* first = stock::create < ember::live_game > ( );
	ember::live_game* second = stock::create < ember::live_game > ( );
	ember::live_game* third = stock::create < ember::live_game > ( );

	if ( report.expect ( ember::live_prepare ( *first, options, false, why ), why.empty ( ) ? "Ember's modules build and start" : why.get ( ) ) ) {

		bool finite = true;

		for ( int32_t t = 0; t < EMBER_LIVE_TICKS; t++ ) {

			ember::live_tick ( *first, lathe::input ( ) );

			if ( t % 100 == 0 ) {

				stock::text where;

				finite = finite && code::live_finite ( *first->in, where );

			}

		}

		uint64_t end = world::snapshot_hash ( *first->in );

		report.expect ( ember_live_number ( *first, "tick" ) == EMBER_LIVE_TICKS && ember_live_number ( *first, "score" ) > 0 && world::world_count ( *first->in ) > 4, "the pilot plays the module game: sparks taken, entities alive" );
		report.expect ( finite, "every number stays finite" );

		options.record = nullptr;

		if ( report.expect ( ember::live_prepare ( *second, options, false, why ), "a second world starts from the built module" ) ) {

			world::replay_check check = world::replay_play ( first->tape, *second->in, second->plan, nullptr );

			report.expect ( check.fine && check.ticks == EMBER_LIVE_TICKS, check.problem.empty ( ) ? "the recording replays with every tick's hash the same" : check.problem.get ( ) );
			report.expect ( world::snapshot_hash ( *second->in ) == end, "and ends in the same world" );

		}

		if ( report.expect ( ember::live_prepare ( *third, options, false, why ), "a third world starts" ) ) {

			for ( int32_t t = 0; t < EMBER_LIVE_TICKS; t++ )
				ember::live_tick ( *third, lathe::input ( ) );

			report.expect ( world::snapshot_hash ( *third->in ) == end, "the same seed and pilot give the same world without the recording" );

		}

	}

	ember::live_release ( *first );
	ember::live_release ( *second );
	ember::live_release ( *third );
	stock::destroy ( first );
	stock::destroy ( second );
	stock::destroy ( third );
	os::folder_remove_tree ( root );

}

void tests::ember_modules_change_while_running ( check& report ) {

	stock::text root;
	stock::text modules;
	stock::text out;

	if ( !ember_live_ready ( "ember_modules_change_while_running", root, modules, out ) )
		return;

	ember::game_options options;
	stock::text why;
	ember::live_game* state = stock::create < ember::live_game > ( );

	options.seeded = true;
	options.seed = 11;
	options.pilot = true;
	options.modules = modules.get ( );
	options.modules_out = out.get ( );

	if ( report.expect ( ember::live_prepare ( *state, options, false, why ), why.empty ( ) ? "Ember's modules build and start" : why.get ( ) ) ) {

		for ( int32_t t = 0; t < 300; t++ )
			ember::live_tick ( *state, lathe::input ( ) );

		int32_t entities = world::world_count ( *state->in );
		int32_t score = ember_live_number ( *state, "score" );
		int32_t tick = ember_live_number ( *state, "tick" );
		code::build_result made;
		bool swapped = false;

		report.expect ( ember_live_swap_text ( stock::path_join ( modules, "rules/rules.cpp" ), "state.score += 10 * state.combo;", "state.score += 1000 * state.combo;" ), "a rule in the running game is changed" );
		report.expect ( code::live_update ( state->live, state->tools, 0, made, swapped ) && swapped && made.compiled == 1, "only the changed file builds, and the module is swapped" );
		report.expect ( world::world_count ( *state->in ) == entities && ember_live_number ( *state, "score" ) == score && ember_live_number ( *state, "tick" ) == tick, "every entity, the score and the tick come through the swap" );

		for ( int32_t t = 0; t < 1200 && ember_live_number ( *state, "score" ) == score; t++ )
			ember::live_tick ( *state, lathe::input ( ) );

		int32_t gained = ember_live_number ( *state, "score" ) - score;

		report.expect ( state->live.settling == LIVE_NONE && state->live.rollbacks == 0, "the first tick with the new code passes its check" );
		report.expect ( gained >= 1000 && gained % 1000 == 0, "the next spark is worth what the new rule says" );

	}

	ember::live_release ( *state );
	stock::destroy ( state );
	os::folder_remove_tree ( root );

}

void tests::ember_live_tests ( suite& into ) {

	into.add ( "ember_modules_replay_identically", ember_modules_replay_identically );
	into.add ( "ember_modules_change_while_running", ember_modules_change_while_running );

}